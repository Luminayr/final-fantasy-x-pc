#!/usr/bin/env python3
"""Copy the decompiled sources into this tree without the parts that only matter for matching the PS2 binary.

usage: python3 tools/import_decomp.py PATH_TO_DECOMP      (run on the branch `decomp`, see README.md)

Takes the committed state (HEAD) of the decomp, never its working files. The result keeps paths and function names, so
that git can merge a later import into the changed port. Removed or changed on the way:
  - EE-only branches (`_R5900`, `VU0_ASM`), with unifdef
  - register pins, empty asm statements and the comments that explain them (DEBT(REG), DEBT(ORDER))
  - an empty asm statement that ties an input to an output becomes the assignment that it is
  - `long`, which has 64 bits on the PS2 and 32 on Windows, becomes `long long`
  - a fixed address that is cast to a pointer goes through EE_ADDR (port/include/ee_hw.h)
  - symbol aliases go through PORT_SYMBOL, because some object formats put an underscore in front of C names, or through
    OVERLAY_SYMBOL if they name something inside an overlay (docs/OVERLAYS.md)
No game data is copied.
"""
import os, re, shutil, subprocess, sys, tarfile, tempfile
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TOPS = ["src/game", "include", "overlays"]
EXTRA = ["LICENSE", "docs/PORTABILITY.md", "docs/VU0.md", "docs/NAMES.md", "docs/EFFECT_SCRIPT.md"]
DROP = {"include/asm_include.h", "include/ee_labels.inc", "include/macro.inc", "include/labels.inc"}
UNIFDEF = ["unifdef", "-U_R5900", "-U__R5900__", "-U__mips__", "-DVU0_ASM=0"]
COMMENT = re.compile(r"/\*.*?\*/", re.S)
NOISE = re.compile(r"[ \t]*/\*\s*DEBT\((?:REG|ORDER)\)(?:(?!\*/).)*\*/", re.S)
TOKEN = re.compile(r'"(?:[^"\\\n]|\\.)*"|\'(?:[^\'\\\n]|\\.)*\'|/\*.*?\*/|//[^\n]*', re.S)
PINNED = re.compile(r'\b(?:register\s+)?([^;{}()=\n]*?\b\w+)\s*(?:__asm__|\basm)\s*\(\s*"\$?(?:[a-z]\d|f?\d+|sp|fp|gp|ra|at|zero)"\s*\)')
PIN = re.compile(r'\s*(?:__asm__|\basm)\s*\(\s*"\$?(?:[a-z]\d|f?\d+|sp|fp|gp|ra|at|zero)"\s*\)')
EMPTY = re.compile(r'\b(?:__asm__|asm)\s*(?:volatile|__volatile__)?\s*\(\s*""')
ALIAS = re.compile(r'\b__asm__\s*\(\s*("[A-Za-z0-9_][\w.+]*")\s*\)')
LONG = re.compile(r"\blong\s+long\b|\blong\b(?!\s+double)")


def closing(text, i):
    """Index of the parenthesis that closes the one at i, skipping string literals."""
    depth, quoted = 0, False
    while True:
        c = text[i]
        if quoted:
            i += c == "\\"
            quoted = c != '"'
        elif c == '"':
            quoted = True
        elif c in "()":
            depth += 1 if c == "(" else -1
            if not depth:
                return i
        i += 1


def split_top(text, sep):
    """Split at sep outside parentheses, brackets and strings."""
    parts, depth, quoted, start = [], 0, False, 0
    for i, c in enumerate(text):
        if c == '"' and text[i - 1:i] != "\\":
            quoted = not quoted
        elif not quoted and c in "([":
            depth += 1
        elif not quoted and c in ")]":
            depth -= 1
        elif not quoted and not depth and c == sep:
            parts.append(text[start:i])
            start = i + 1
    return parts + [text[start:]]


def tied_copies(body):
    """An empty asm statement copies an input to the output that it is tied to: asm("" : "=r"(a) : "0"(b)) is a = b."""
    parts = split_top(body, ":")
    operand = lambda s: re.match(r'\s*"([^"]*)"\s*\((.*)\)\s*$', s, re.S)
    outs = [operand(o) for o in split_top(parts[1], ",")] if len(parts) > 1 else []
    copies = []
    for m in map(operand, split_top(parts[2], ",") if len(parts) > 2 else []):
        if m and m[1].isdigit() and outs[int(m[1])][2].strip() != m[2].strip():
            copies.append(f"{outs[int(m[1])][2].strip()} = {m[2].strip()}")
    return copies


def drop_empty_asm(text):
    out, pos = [], 0
    for m in EMPTY.finditer(text):
        if m.start() < pos:
            continue
        begin = text.index("(", m.start())
        end = closing(text, begin) + 1
        copies = tied_copies(text[begin + 1:end - 1])
        if copies:
            out += [text[pos:m.start()], copies[0] if len(copies) == 1 else "(" + ", ".join(copies) + ")"]
            pos = end
            continue
        tail = re.compile(r"[ \t]*;").match(text, end)
        before = COMMENT.sub("", text[max(0, m.start() - 400):m.start()]).rstrip(" \t\n\\")
        out.append(text[pos:m.start()])
        if tail and before[-1:] in (";", "{", "}", ":", ""):
            pos = tail.end()
            line = "".join(out)
            start = line.rfind("\n") + 1
            rest = re.compile(r"[ \t]*(?:/\*(?:(?!\*/)[^\n])*\*/)?[ \t]*\n").match(text, pos)
            if not line[start:].strip() and rest and before[-1:] != ":":      # the statement had a line of its own
                out, pos = [line[:start]], rest.end()
            elif before[-1:] == ":":
                out.append(";")
        else:
            out.append("(void)0")
            pos = end
    return "".join(out) + text[pos:]


def widen_long(text):
    parts, pos = [], 0
    for m in TOKEN.finditer(text):      # not in strings and comments
        parts += [LONG.sub("long long", text[pos:m.start()]), m[0]]
        pos = m.end()
    return "".join(parts) + LONG.sub("long long", text[pos:])


def fixed_addresses(text):
    """A number cast to a pointer is a place in the memory of the PS2: (T *)0x70000000 becomes (T *)EE_ADDR(0x70000000)."""
    def cast(code):
        out, pos = [], 0
        for m in re.finditer(r"\)\s*(\(?\s*)(0x[0-9A-Fa-f]{6,8})(?:U|L|UL)?\b", code):
            depth, i = 0, m.start()
            while i >= 0:
                depth += (code[i] == ")") - (code[i] == "(")
                if not depth:
                    break
                i -= 1
            address = int(m[2], 16)
            if i < 0 or not re.search(r"\*\s*(?:volatile\s*)?\)|\(\s*\*", code[i:m.start() + 1]):
                continue
            if re.search(r"[\w\])]\s*$", code[:i]) and not re.search(r"\breturn\s*$", code[:i]):      # a call, not a cast
                continue
            if 0x100000 <= address < 0x10000000 or address >> 16 in (0x1000, 0x1100, 0x1200, 0x7000):
                out += [code[pos:m.start(2)], f"EE_ADDR({m[2]})"]
                pos = m.end()
        return "".join(out) + code[pos:]

    parts, pos = [], 0
    for m in TOKEN.finditer(text):      # not in strings and comments
        parts += [cast(text[pos:m.start()]), m[0]]
        pos = m.end()
    return "".join(parts) + cast(text[pos:])


def convert(text):
    text = drop_empty_asm(text)
    text = re.sub(r"\bregister\s+(?=[^;]*?(?:__asm__|\basm)\s*\()", "", text)
    text = PIN.sub("", text)
    text = NOISE.sub("", text)
    text = re.sub(ALIAS.pattern.replace('"[A-Za-z0-9_]', '"(?:D|func)_01B', 1), r"__asm__(OVERLAY_SYMBOL(\1))", text)
    text = re.sub(r"__asm__\((SYM_\w+)\)", r"__asm__(OVERLAY_SYMBOL(\1))", text)      # update_ribbon_battle_scene.inc.c
    text = ALIAS.sub(r"__asm__(PORT_SYMBOL(\1))", text)
    text = widen_long(text)
    text = fixed_addresses(text)
    text = re.sub(r"[ \t]+\n", "\n", text)
    return re.sub(r"\n{4,}", "\n\n\n", text)


def port_owned():
    """Only port branches have this list. The generated branch imports every file."""
    path = os.path.join(ROOT, "PORT_OWNED")
    if not os.path.exists(path):
        return set()
    with open(path, encoding="utf-8") as lines:
        return {line.strip() for line in lines if line.strip()}


def clear_import(directory, owned):
    """Leave port files in place, including those removed upstream."""
    if directory in owned:
        return
    path = os.path.join(ROOT, directory)
    if os.path.islink(path) or not os.path.isdir(path):
        if os.path.lexists(path):
            os.unlink(path)
    elif any(f.startswith(directory + "/") for f in owned):
        for name in os.listdir(path):
            clear_import(directory + "/" + name, owned)
    else:
        shutil.rmtree(path)


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    owned = port_owned()
    decomp = os.path.abspath(sys.argv[1])
    git = lambda *a: subprocess.run(["git", "-C", decomp, *a], check=True, capture_output=True, text=True).stdout.strip()
    commit = git("rev-parse", "HEAD")
    with tempfile.TemporaryDirectory() as tmp:
        tar = os.path.join(tmp, "x.tar")
        git("archive", "-o", tar, "HEAD", *TOPS, *EXTRA)
        with tarfile.open(tar) as t:
            t.extractall(tmp, filter="data")
        os.remove(tar)
        files = [os.path.relpath(os.path.join(d, n), tmp) for d, _, names in os.walk(tmp) for n in names]
        files = sorted(f for f in files if f not in DROP and f not in owned and (f in EXTRA or f.endswith((".c", ".h", ".inc", ".md"))))

        def one(f):
            path = os.path.join(tmp, f)
            data = open(path, encoding="utf-8", errors="surrogateescape").read()
            if f.endswith((".c", ".h", ".inc")):
                if re.search(r"^[ \t]*#.*(?:R5900|VU0_ASM|__mips__)", data, re.M):
                    r = subprocess.run([*UNIFDEF, path], capture_output=True)
                    if r.returncode > 1:
                        return f, None, r.stderr.decode()
                    data = r.stdout.decode("utf-8", "surrogateescape")
                data = convert(data)
                if f == "include/common.h":
                    data = data.replace('#include "asm_include.h"', '#include "port_symbol.h"')
            return f, data, ""

        with ThreadPoolExecutor(8) as pool:
            done = list(pool.map(one, files))
    bad = [(f, e) for f, d, e in done if d is None]
    if bad:
        sys.exit("\n".join(f"{f}: {e}" for f, e in bad))
    for top in TOPS:
        clear_import(top, owned)
    for f, data, _ in done:
        os.makedirs(os.path.dirname(os.path.join(ROOT, f)) or ROOT, exist_ok=True)
        with open(os.path.join(ROOT, f), "w", encoding="utf-8", errors="surrogateescape") as out:
            out.write(data)
    with open(os.path.join(ROOT, "UPSTREAM"), "w") as out:
        out.write(f"https://github.com/khasinski/final-fantasy-x-decomp\n{commit}\n")
    print(f"{len(done)} files from {commit[:9]}")


if __name__ == "__main__":
    main()
