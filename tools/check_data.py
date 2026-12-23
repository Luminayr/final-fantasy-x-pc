#!/usr/bin/env python3
"""Compare the converted data with the original executable, through the game's own declarations.

usage: python3 tools/check_data.py BUILD_DIR PATH_TO_DECOMP [--scan FILE]      (after tools/gen_data.py and a build in BUILD_DIR)

For each source file that sees declared variables, this writes a C file into BUILD_DIR/../data_check that includes the source
file and reads each variable the way C does: member by member, with the layout of the host compiler. Numbers must have the
bytes of the executable. A pointer must lead to the symbol, or the member of a symbol, that the original address names. All of
it is linked with the rest of the game; functions that do not exist yet become stubs."""
import collections, glob, hashlib, os, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import gen_data
from gen_data import BSS, DATA, Object

FLAGS = "-std=gnu89 -fsigned-char -fwrapv -fno-strict-aliasing -fno-builtin -w -Wno-return-mismatch -g0 -O0".split()
MAIN = r'''
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "check.h"

typedef struct { unsigned ee; const char *symbol; unsigned offset; } Target;
extern const Target checkTargets[];
extern const unsigned checkTargetCount;
static unsigned char *s_File;
static long s_Numbers, s_Bytes, s_Pointers, s_Nulls, s_Places, s_Bad;

static void bad(const char *what, unsigned ee, const char *text)
{
    if (s_Bad++ < 40) {
        printf("BAD %s at 0x%X: %s\n", what, ee, text);
    }
}

static const unsigned char *original(unsigned ee)
{
    static const unsigned char zero[0x200000];
    return ee >= 0x300500 && ee < 0x57CB0C ? s_File + ee - 0xFF000 : zero;
}

void checkNumber(unsigned ee, const void *host, unsigned long long size, unsigned eeSize, const char *text)
{
    s_Numbers++;
    s_Bytes += eeSize;
    if (size != eeSize) {
        bad("size", ee, text);
    } else if (memcmp(host, original(ee), size) != 0) {
        bad("number", ee, text);
    }
}

void checkPointer(unsigned ee, const void *value, unsigned long long size, const char *text)
{
    unsigned word, low = 0, high = checkTargetCount;

    memcpy(&word, original(ee), 4);
    if (size != 8) {
        bad("pointer size", ee, text);
    }
    if (word < 0x100000 || word >= 0x10000000) {
        s_Nulls++;
        if ((unsigned long long)value != word && value != ffxHostAddress(word)) {      /* registers have storage */
            bad("null or number", ee, text);
        }
        return;
    }
    s_Pointers++;
    while (low < high) {
        unsigned middle = (low + high) / 2;
        if (checkTargets[middle].ee < word) {
            low = middle + 1;
        } else {
            high = middle;
        }
    }
    if (low == checkTargetCount || checkTargets[low].ee != word) {
        bad("unknown target", ee, text);
    } else if (value != checkTargets[low].symbol + checkTargets[low].offset) {
        bad("pointer", ee, text);
    }
}

/* A member of a variable is where the tables say, and the address goes both ways. */
void checkPlace(unsigned ee, const void *host, const void *base, unsigned offset, const char *text)
{
    s_Places++;
    if ((const char *)host - (const char *)base != offset) {
        bad("offset", ee, text);
    }
    if (ffxHostAddress(ee) != host) {
        bad("ffxHostAddress", ee, text);
    }
    if (ffxEeAddress(host) != ee) {
        bad("ffxEeAddress", ee, text);
    }
}

void checkSize(unsigned ee, unsigned long long size, unsigned expected, const char *text)
{
    if (size != expected) {
        bad("size", ee, text);
    }
}

int main(int argc, char **argv)
{
    FILE *f = fopen(argv[1], "rb");
    const char *error;
    long size;

    fseek(f, 0, SEEK_END);
    size = ftell(f);
    rewind(f);
    s_File = malloc(size);
    if (fread(s_File, 1, size, f) != (size_t)size) {
        return 2;
    }
    s_File[size / 2] ^= 1;
    if (!ffxLoadExecutable(s_File, size)) {
        bad("SHA1", 0, "a changed file is accepted");
    }
    s_File[size / 2] ^= 1;
    if ((error = ffxLoadExecutable(s_File, size)) != 0) {
        puts(error);
        return 2;
    }
    checkAll();
    printf("%ld numbers and blocks of numbers (%ld bytes), %ld pointers, %ld null or number in a pointer, %ld places: %ld wrong\n",
           s_Numbers, s_Bytes, s_Pointers, s_Nulls, s_Places, s_Bad);
    return s_Bad != 0;
}
'''
HEADER = '''#pragma once
#include "ee_data.h"
void checkNumber(unsigned ee, const void *host, unsigned long long size, unsigned eeSize, const char *text);
void checkPointer(unsigned ee, const void *value, unsigned long long size, const char *text);
void checkPlace(unsigned ee, const void *host, const void *base, unsigned offset, const char *text);
void checkSize(unsigned ee, unsigned long long size, unsigned expected, const char *text);
void checkAll(void);
#define N(ee, size, x) checkNumber(ee, &(x), sizeof(x), size, #x);
#define A(ee, size, count, x) checkNumber(ee, &(x), sizeof((x)[0]) * (count), size, #x);
#define P(ee, x) checkPointer(ee, (const void *)(unsigned long long)(x), sizeof(x), #x);
#define O(ee, offset, base, x) checkPlace(ee, &(x), &(base), offset, #x);
#define S(ee, size, x) checkSize(ee, sizeof(x), size, #x);
'''


class Lines:
    """Checks for one declaration."""
    def __init__(self, l):
        self.l, self.out, self.skipped = l, [], 0

    def walk(self, t, x, ee, host, base, contents, place):
        l = self.l
        if not l.wide(t):
            if l.size(t):
                if contents:
                    self.out.append(f"N({ee:#x}, {l.size(t):#x}, {x})")
                if place:
                    self.out.append(f"O({ee:#x}, {host:#x}, {base}, {x})")
        elif t[0] in "pn":
            if contents:
                self.out.append(f"P({ee:#x}, {x})")
            if place:
                self.out.append(f"O({ee:#x}, {host:#x}, {base}, {x})")
        elif t[0] == "a":
            for i in range(max(t[1], 0)):
                edge = place and i in (0, t[1] - 1)
                if contents or edge:
                    self.walk(t[2], f"{x}[{i}]", ee + i * l.size(t[2]), host + i * l.size(t[2], True), base, contents, edge)
        else:
            r = l.ee[t[1]]
            for (name, _, f, bits), (_, eo, ho, _), h in zip(r["fields"], l.fields(t[1]), l.host[t[1]]["fields"]):
                if name.startswith("pad") and f != h[2]:      # filler that follows another structure
                    continue
                if bits:
                    self.skipped += 1
                    continue
                path = f"{x}.{name}" if re.match(r"\w+$", name) else x
                if r["union"] and contents and not (r["size"] == 4 and l.wide(f)):
                    self.skipped += 1      # one word of a union is checked as the address that it can be
                    continue
                if not r["union"] or l.wide(f):
                    self.walk(f, path, ee + eo, host + ho, base, contents, place)
                    if r["union"]:      # the tables describe a union by its first member with an address
                        place = False


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    scan = sys.argv[sys.argv.index("--scan") + 1] if "--scan" in sys.argv else None
    if scan:
        args.remove(scan)
    build, decomp = map(os.path.abspath, args)
    g = gen_data.Generator(decomp, scan and os.path.abspath(scan))
    g.place()
    g.check()
    out = os.path.join(os.path.dirname(build), "data_check")
    os.makedirs(out, exist_ok=True)
    for f in glob.glob(out + "/*.[co]"):
        os.remove(f)
    write = lambda n, s: open(os.path.join(out, n), "w").write(s)
    files, seen, stats = collections.defaultdict(list), set(), collections.Counter()
    checked = set()
    for label, name, t, local, path in g.places:
        if label not in g.classes or g.classes[label] == "elsewhere":
            continue
        if local:
            continue
        ee = g.address(label)
        key = (label, repr(t))
        if key in seen:
            continue
        seen.add(key)
        checked.add(label)
        lines = Lines(g.l)
        open_array = t[0] == "a" and t[1] < 0
        t = g.sized(t, ee)
        settled = g.find(ee)
        if settled and t[0] == "a":      # an array without a size: as many elements as the object has
            t = ["a", min(t[1], (settled.address + settled.size - ee) // max(g.l.size(t[2]), 1)), t[2]]
        contents = DATA <= ee < BSS
        if open_array and not g.l.wide(t):
            if contents and t[1]:
                lines.out.append(f"A({ee:#x}, {g.l.size(t):#x}, {t[1]}, {name})")
            lines.out.append(f"O({ee:#x}, 0, {name}, {name})")
        else:
            lines.walk(t, name, ee, 0, name, contents, True)
        stats["members not checked: bit-fields and unions"] += lines.skipped
        files[path] += lines.out
    objects = []
    for i, (path, lines) in enumerate(sorted(files.items())):
        # a C compiler is slow with very long functions
        parts = [lines[j:j + 2000] for j in range(0, len(lines), 2000)]
        body = "".join(f"static void check{i}_{j}(void)\n{{\n" + "\n".join(p) + "\n}\n" for j, p in enumerate(parts))
        calls = "\n".join(f"    check{i}_{j}();" for j in range(len(parts)))
        write(f"check{i}.c", f'#include "{os.path.join(ROOT, path)}"\n#include "check.h"\n{body}void check{i}(void)\n{{\n{calls}\n}}\n')
        objects.append((path, f"check{i}"))
    write("check.h", HEADER)
    write("check_all.c", "".join(f"void check{i}(void);\n" for i in range(len(files))) + "void checkAll(void)\n{\n" +
          "".join(f"    check{i}();\n" for i in range(len(files))) + "}\n")
    write("check_main.c", MAIN)
    targets = {}
    for o in g.objects:
        for eo, _, _, k in o.runs:
            v = g.word(o.address + eo) if k == "P" else 0
            if not 0x100000 <= v < 0x10000000 or v in targets:
                continue
            t = g.find(v)
            at_label = next((n for n, a in g.image.items() if a == v), None) if not t else None
            targets[v] = (g.functions[v], 0) if v in g.functions else (t.name, t.place(v - t.address)) if t else \
                (at_label, 0) if at_label else ("ffxImage", v)
            stats["targets: " + ("function" if v in g.functions else "member of a converted object" if t and v != t.address else
                                 "converted object" if t else "variable in the image" if at_label else "unnamed place in the image")] += 1
    names = sorted({n for n, _ in targets.values()})
    write("check_targets.c", '#include "common.h"\n' + "".join(f"extern char T{i}[] __asm__(PORT_SYMBOL(\"{n}\"));\n" for i, n in enumerate(names)) +
          "const struct { unsigned ee; const char *symbol; unsigned offset; } checkTargets[] = {\n" +
          "".join(f"    {{ {v:#x}, T{names.index(n)}, {o:#x} }},\n" for v, (n, o) in sorted(targets.items())) +
          f"}};\nconst unsigned checkTargetCount = {len(targets)};\n")
    includes = [f"-I{out}"] + [f"-I{os.path.join(ROOT, d)}" for d in ("port/include", "include", "overlays", "src")]

    def compile(name):
        r = subprocess.run(["clang", *FLAGS, *includes, "-c", f"{out}/{name}.c", "-o", f"{out}/{name}.o"], capture_output=True, text=True)
        return name, r.stderr if r.returncode else ""

    own = [n for _, n in objects] + ["check_all", "check_main", "check_targets"]
    with ThreadPoolExecutor(6) as pool:
        errors = [(n, e) for n, e in pool.map(compile, own) if e]
    for n, e in errors[:10]:
        print(n, e[:600])
    if errors:
        sys.exit(f"{len(errors)} files do not compile")
    replaced = {p for p, _ in objects}
    ext = ".o" if glob.glob(build + "/**/*.c.o", recursive=True) else ".obj"
    game = [f for f in glob.glob(f"{build}/CMakeFiles/game.dir/**/*{ext}", recursive=True)
            if os.path.relpath(f, build + "/CMakeFiles/game.dir").removesuffix(ext) not in replaced]
    link = [f"{out}/{n}.o" for n in own] + game + glob.glob(f"{build}/CMakeFiles/gamedata.dir/**/*{ext}", recursive=True)
    r = subprocess.run(["clang", "-c", "-x", "c", "/dev/null", "-o", f"{out}/stubs.o"])
    cmd = ["clang", *link, f"{out}/stubs.o", "-o", f"{out}/data_check"] + ([] if sys.platform == "darwin" else ["-lm"])
    r = subprocess.run(cmd + (["-Wl,-undefined,error"] if sys.platform == "darwin" else []), capture_output=True, text=True)
    missing = sorted(set(re.findall(r'^  "_([^"]+)", referenced from', r.stderr, re.M)) | set(re.findall(r"undefined (?:reference to|symbol:) [`']?([\w.+]+)", r.stderr)))
    data = [m for m in missing if m in g.decls and g.classes.get(m) != "elsewhere"]
    if data:
        print("data without a definition:", ", ".join(data))
    write("stubs.c", '#include "common.h"\n' + "".join(f"void stub{i}(void) __asm__(PORT_SYMBOL(\"{n}\"));\nvoid stub{i}(void) {{ __builtin_trap(); }}\n"
                                                      for i, n in enumerate(missing)))
    print(compile("stubs")[1], end="")
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode:
        sys.exit(r.stderr[:3000])
    print(f"{len(checked)} variables checked in {len(files)} files, {len(missing)} stubs for missing functions")
    declared = {l for l, c in g.classes.items() if c not in ("elsewhere", "found")}
    print("not checked, declared inside a function or in a file that clang does not compile yet:", ", ".join(sorted(declared - checked)) or "none")
    for k, v in sorted(stats.items()):
        print(f"  {k}: {v}")
    sys.exit(subprocess.run([f"{out}/data_check", os.path.join(decomp, "baserom/SCES_504.90")]).returncode)


if __name__ == "__main__":
    main()
